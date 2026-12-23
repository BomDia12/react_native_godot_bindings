import {QueryClient, QueryClientProvider, useMutation, useQuery, useQueryClient} from '@tanstack/react-query';
import {Text, View} from 'react-native';
import {Button} from './controls';

const client = new QueryClient({defaultOptions: {queries: {retryDelay: 50}}});
const requests = {scores: 0, add: 0};
globalThis.__query = {requests};

const scores = [10, 20];
const respond = value => new Promise(resolve => setTimeout(() => resolve(value), 50));

async function fetchScores() {
  requests.scores++;
  if (requests.scores === 1) {
    await respond();
    throw new Error('The first request fails');
  }
  return respond([...scores]);
}

async function addScore(score) {
  requests.add++;
  scores.push(score);
  return respond();
}

function Total() {
  const {data, isPending} = useQuery({queryKey: ['scores'], queryFn: fetchScores});
  return <Text testID="total">{isPending ? 'loading' : data.reduce((sum, score) => sum + score)}</Text>;
}

function Best() {
  const {data} = useQuery({queryKey: ['scores'], queryFn: fetchScores, select: values => Math.max(...values)});
  return <Text testID="best">{data ?? 'loading'}</Text>;
}

function AddScore() {
  const queryClient = useQueryClient();
  const {mutate} = useMutation({
    mutationFn: addScore,
    onSuccess: () => queryClient.invalidateQueries({queryKey: ['scores']}),
  });
  return <Button testID="add" title="Add a score" onPress={() => mutate(30)} />;
}

export default function Query() {
  return (
    <QueryClientProvider client={client}>
      <View>
        <Total />
        <Best />
        <AddScore />
      </View>
    </QueryClientProvider>
  );
}
